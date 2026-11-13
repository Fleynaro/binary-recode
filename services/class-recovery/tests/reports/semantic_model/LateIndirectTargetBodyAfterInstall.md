# LateIndirectTargetBodyAfterInstall

The function body matching the pending CALLIND address is now installed. The analysis session resolves its field use without replacing the caller's local graph.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `late-indirect-body-v1` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 7 / 10 |
| Symbolic implicit-entry ports | 1 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 1 / 0 |
| Relations / fields / type uses / frontiers | 13 / 2 / 10 / 1 |
| Source instructions / exact encodings / observed bytes | 4 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `late_body_dispatch_caller` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `late_body_field_target` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `late_body_dispatch_caller` at `ram:0x929000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `late_body_field_target` at `ram:0x92a000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Indirect-call target discovery and value route

This section records bounded local reaching-store and image evidence used to evaluate indirect call targets. Read-only permissions and relocation formulas are evidence about the captured image, not proof that the runtime memory can never change. Every candidate keeps a residual unknown alternative unless the analyzer can prove a closed target set.

| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | Expression complete |
|---|---|---|---:|---|---|
| F0/O2 | late_body_field_target | `ram:0x92a000` | 1 | yes | yes |

| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |
|---|---|---|---:|---:|---|---|---|---|

```mermaid
flowchart LR
  %% CALLIND sites and their alternatives are evenly sampled to the report row limit; full counts remain in the model.
  STATIC_CALL_0(["CALLIND F0/O2"])
  STATIC_FLOW_0_0["late_body_dispatch_caller/O1 / COPY"]
  STATIC_FLOW_0_1["late_body_dispatch_caller/O2 / CALLIND"]
  STATIC_FLOW_0_0 -->|indirect target / must| STATIC_FLOW_0_1
  STATIC_TARGET_0_0(["ram:0x92a000"])
  STATIC_TARGET_0_0 --> STATIC_CALL_0
  STATIC_UNKNOWN_0(["residual unknown target"])
  STATIC_CALL_0 -.-> STATIC_UNKNOWN_0
```

## Function late_body_dispatch_caller

Entry: `ram:0x929000`; graph revision: 1; operations: 3; values: 3.

### Independent source-model oracle

```c
void dispatch_if_available(Object *object) { call_indirect(0x92a000, object); }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x929000 | 0 | COPY | register:0x0:8 | const:0x92a000:8 |
| ram:0x929001 | 0 | CALLIND | - | register:0x0:8 |
| ram:0x929002 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function late_body_field_target

Entry: `ram:0x92a000`; graph revision: 2; operations: 4; values: 7.

### Independent source-model oracle

```c
unsigned int late_method(Object *object) { return object->field_0x20; }
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x92a000 | 0 | INT_ADD | unique:0x92a100:8 | register:0x8:8, const:0x20:8 |
| ram:0x92a000 | 1 | LOAD | unique:0x92a108:4 | const:0x1:8, unique:0x92a100:8 |
| ram:0x92a000 | 2 | COPY | register:0x0:4 | unique:0x92a108:4 |
| ram:0x92a000 | 3 | RETURN | - | const:0x0:8 |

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
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O11 (F1/V2), O12 (F1/V3) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 1 | O11, O12 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |
| G2 | 32 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | may | prior row #0 / original machine field #0 / source guard context C0 `true` via call O2 / actual O9223372036854775825 / delta 0 |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0, G2 | 1 | yes | +0x20/4B / R | F0, F1 |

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
| `O13 (late_body_field_target / V4)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O13 (late_body_field_target / V4)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O10 (late_body_field_target / V1)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O10 (late_body_field_target / V1)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O3 (late_body_dispatch_caller / V1)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (late_body_dispatch_caller / op2)` |
| `O10 (late_body_field_target / V1)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O17 (late_body_dispatch_caller / V9223372036854775825)` | data pointer | 64 bits | whole value | upper requirement | none | may | C1 / `callsite(psm-function-sha256-v1-5a8d9a95b56d025744ca2fb9fe98b9a11588229c9b239a7a3e256b3d3262cfdf,op=2) && (true)` | `O1 (late_body_dispatch_caller / op2)` |
| `O13 (late_body_field_target / V4)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `true` | `O7 (late_body_field_target / op2)` |
| `O17 (late_body_dispatch_caller / V9223372036854775825)` | data pointer | 64 bits | whole value | upper requirement | read pointee | may | C1 / `callsite(psm-function-sha256-v1-5a8d9a95b56d025744ca2fb9fe98b9a11588229c9b239a7a3e256b3d3262cfdf,op=2) && (true)` | `O1 (late_body_dispatch_caller / op2)` |
| `O4 (late_body_dispatch_caller / V2)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O0 (late_body_dispatch_caller / op1)` |

## Invocation-context field views

Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative view of a callee field. A view may continue through several call boundaries; each row represents one callsite, retains its immediate source row, and ultimately points to the same original machine operation. Caller invocation context and the original field guard are printed separately because their predicates belong to different function scopes; a composite context below links them with an explicit AND edge. Projected certainty never exceeds either supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes remain unprojected.

| Source field row and object view | Caller field row and view | Call binding | Invocation context |
|---|---|---|---|
| field #0 / local observation / late_body_field_target / G0 +0x20 / 4 bytes / operation late_body_field_target O2 / constant address / original guard C0 `true` | field #1 / late_body_dispatch_caller / G2 +0x20 / 4 bytes (delta +0x0, may; constant address; context C3: true) | late_body_dispatch_caller O9223372036854775825 -> late_body_field_target O4 | C1 / late_body_dispatch_caller / `callsite(psm-function-sha256-v1-5a8d9a95b56d025744ca2fb9fe98b9a11588229c9b239a7a3e256b3d3262cfdf,op=2) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | O13 | - | - | No typed atoms | - | - | - | - |

## Conjunctive context compositions

Each row is one required AND edge. Child contexts retain their own function-local SSA and CFG namespace; `alternative_contexts` remains a separate OR relation. Follow every child context to its typed guard rows above.

| Projected context | Required child | Child function scope | Child predicate |
|---:|---:|---|---|
| C3 | C0 | late_body_field_target / F1 | `true` |
| C3 | C1 | late_body_dispatch_caller / F0 | `callsite(psm-function-sha256-v1-5a8d9a95b56d025744ca2fb9fe98b9a11588229c9b239a7a3e256b3d3262cfdf,op=2) && (true)` |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.


## Symbolic function input ports

These semantic endpoints preserve exact caller-entry storage when Global DFG has no local SSA value node. Their identities belong to this semantic model and do not fabricate local graph IDs.

| Semantic node | Function | Exact storage |
|---|---|---|
| O17 | F0 | `register:0x8:8` |
```mermaid
flowchart LR
  O3["F0 / V1"]
  O4["F0 / V2"]
  O10["F1 / V1"]
  O11["F1 / V2"]
  O12["F1 / V3"]
  O13["F1 / V4"]
  O14["F1 / V5"]
  O15["F1 / V6"]
  O17["F0 / implicit input register:0x8:8"]
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O10
  O4 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O3
  O13 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O14 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O6| O10
  O15 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O11
  O10 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O7| O11
  O11 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O8| O12
  O17 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O13
  O17 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O13
  O17 -.->|same object / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O13
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O7| O10
  O13 -->|address expression / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O10
  O13 -->|subobject / delta +32 bytes / address calculation / unspecified to unspecified / c0 / boundary O6| O10
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 0 | `true` | must | 7 |
| exact bits | exact identity | O4 | [0,64) | O3 | [0,64) | - | `true` | must | 0 |
| computed dependency | address calculation | O13 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | address calculation | O14 | unspecified | O10 | unspecified | - | `true` | may | 6 |
| computed dependency | memory load | O15 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| computed dependency | memory load | O10 | unspecified | O11 | unspecified | - | `true` | may | 7 |
| exact bits | exact identity | O11 | [0,32) | O12 | [0,32) | - | `true` | must | 8 |
| call argument | call argument transfer | O17 | [0,64) | O13 | [0,64) | 1 | `true` | may | 1 |
| exact bits | call argument transfer | O17 | [0,64) | O13 | [0,64) | 1 | `true` | may | 1 |
| same object | call argument transfer | O17 | [0,64) | O13 | [0,64) | 1 | `true` | may | 1 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 0 | `true` | must | 7 |
| address expression / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 0 | `true` | must | 6 |
| subobject / delta +32 bytes | address calculation | O13 | unspecified | O10 | unspecified | 0 | `true` | must | 6 |

## Independent machine oracle

### MUST

- The CALLIND target resolves to the newly installed function body.
- The target's four-byte read at +0x20 is grounded in its Low P-code.

### MAY

- The same caller graph revision remains installed across target-body arrival.

### MUST NOT

- The new target requires replacement of the unchanged caller graph.

## Unresolved frontiers

- **call_target_residual_unknown** at `late_body_dispatch_caller/O2` / context C1: The call has an unresolved target alternative; known targets remain indexed separately.
