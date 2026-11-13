# S3_3OpaqueCallbackCallsiteUnknownBoundary

An opaque registration routine receives the same callback with two different object contexts. Without an environment relation, neither registration is connected to the callback body or a later event dispatcher.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `S3.3_opaque_callback_registry` |
| Global DFG target epoch | 1 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 3 / 18 / 25 |
| Symbolic implicit-entry ports | 0 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 0 / 0 |
| Relations / fields / type uses / frontiers | 17 / 1 / 15 / 3 |
| Source instructions / exact encodings / observed bytes | 15 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `opaque_event_dispatch_machine` | 0 / 3 | 0 B | partial | `unavailable` | 0 |
| `opaque_callback_registry_registration_machine` | 0 / 9 | 0 B | partial | `unavailable` | 0 |
| `registered_callback_machine` | 0 / 3 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `opaque_event_dispatch_machine` at `ram:0xf62000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `opaque_callback_registry_registration_machine` at `ram:0xf61000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `registered_callback_machine` at `ram:0xf63000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function opaque_callback_registry_registration_machine

Entry: `ram:0xf61000`; graph revision: 1; operations: 9; values: 11.

### Independent source-model oracle

```c
struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };
void fx_register_callback(fx_CallbackUser *p, fx_CallbackUser *q) {
    external_register(fx_registered_callback, p);
    external_register(fx_registered_callback, q);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf61000 | 0 | COPY | unique:0xf61100:8 | register:0x8:8 |
| ram:0xf61001 | 0 | COPY | unique:0xf61108:8 | register:0x10:8 |
| ram:0xf61002 | 0 | COPY | register:0x8:8 | const:0xf63000:8 |
| ram:0xf61003 | 0 | COPY | register:0x10:8 | unique:0xf61100:8 |
| ram:0xf61004 | 0 | CALL | - | const:0xf71000:8 |
| ram:0xf61005 | 0 | COPY | register:0x8:8 | const:0xf63000:8 |
| ram:0xf61006 | 0 | COPY | register:0x10:8 | unique:0xf61108:8 |
| ram:0xf61007 | 0 | CALL | - | const:0xf71000:8 |
| ram:0xf61008 | 0 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F0([function entry])
  B_F0_1["block 1"]
  B_F0_2["block 2"]
  B_F0_3["block 3"]
  ENTRY_F0 -->|entry e1| B_F0_1
  B_F0_1 -->|e2 / unconditional| B_F0_2
  B_F0_2 -->|e3 / unconditional| B_F0_3
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 2 | `true` | no |
| 3 | 2 | 3 | `true` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|

## Function opaque_event_dispatch_machine

Entry: `ram:0xf62000`; graph revision: 2; operations: 3; values: 4.

### Independent source-model oracle

```c
void fx_dispatch_external_event(unsigned int event) {
    external_dispatch(event); // May invoke a registered callback later.
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf62000 | 0 | COPY | unique:0xf62080:4 | register:0x8:4 |
| ram:0xf62001 | 0 | CALL | - | const:0xf72000:8 |
| ram:0xf62002 | 0 | RETURN | - | const:0x0:8 |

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

## Function registered_callback_machine

Entry: `ram:0xf63000`; graph revision: 3; operations: 6; values: 10.

### Independent source-model oracle

```c
struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };
void fx_registered_callback(fx_CallbackUser *context, unsigned int event) {
    if (event == 1) observe64(context->payload);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xf63000 | 0 | INT_EQUAL | unique:0xf63100:1 | register:0x10:4, const:0x1:4 |
| ram:0xf63000 | 1 | CBRANCH | - | const:0xf63003:8, unique:0xf63100:1 |
| ram:0xf63001 | 0 | RETURN | - | const:0x0:8 |
| ram:0xf63003 | 0 | INT_ADD | unique:0xf63108:8 | register:0x8:8, const:0x8:8 |
| ram:0xf63003 | 1 | LOAD | unique:0xf63110:8 | const:0x1:8, unique:0xf63108:8 |
| ram:0xf63003 | 2 | RETURN | - | const:0x0:8 |

### Local CFG

```mermaid
flowchart TD
  ENTRY_F2([function entry])
  B_F2_1["block 1"]
  B_F2_2["block 2"]
  B_F2_3["block 3"]
  ENTRY_F2 -->|entry e1| B_F2_1
  B_F2_1 -->|e2 / guarded| B_F2_3
  B_F2_1 -->|e3 / guarded| B_F2_2
```

| Edge | Source | Destination | Guard | Back edge |
|---:|---:|---:|---|---|
| 1 | entry | 1 | `true` | no |
| 2 | 1 | 3 | `register:16:4 == const:1:4` | no |
| 3 | 1 | 2 | `register:16:4 != const:1:4` | no |

### Memory observations

| Access | Operation | Width | Kind | Normalized offset | Unknown effect |
|---:|---:|---:|---|---:|---|
| 1 | 5 | 8 bytes | read | 8 | no |

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O3 (F0/V1), O4 (F0/V2) |
| 1 | O16 (F1/V1), O19 (F1/V4), O22 (F1/V7) |
| 2 | O17 (F1/V2), O21 (F1/V6), O23 (F1/V8) |
| 3 | O18 (F1/V3), O20 (F1/V5), O24 (F1/V9) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O3, O4 | `copy.same-width.bits.v1` |
| 1 | O16, O19, O22 | `copy.same-width.bits.v1` |
| 2 | O17, O21, O23 | `copy.same-width.bits.v1` |
| 3 | O18, O20, O24 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. The physical contiguous interval remains available for existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 8 | 8 bytes | whole access |  | read | unknown (no typed use) | `(true && register:16:4 == const:1:4)` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x8/8B / R | F0 |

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
| `O40 (registered_callback_machine / V8)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O40 (registered_callback_machine / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O34 (registered_callback_machine / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O34 (registered_callback_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | none | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O33 (registered_callback_machine / V1)` | boolean | 8 bits | whole value | lower alternative | none | must | - | `O27 (registered_callback_machine / op1)` |
| `O36 (registered_callback_machine / V4)` | integer | 32 bits | whole value | upper requirement | none | must | - | `O27 (registered_callback_machine / op1)` |
| `O33 (registered_callback_machine / V1)` | boolean | 8 bits | whole value | upper requirement | none | must | - | `O28 (registered_callback_machine / op2)` |
| `O5 (opaque_event_dispatch_machine / V3)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O1 (opaque_event_dispatch_machine / op2)` |
| `O25 (opaque_callback_registry_registration_machine / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O11 (opaque_callback_registry_registration_machine / op5)` |
| `O25 (opaque_callback_registry_registration_machine / V10)` | code pointer | unspecified | whole value | upper requirement | none | must | - | `O14 (opaque_callback_registry_registration_machine / op8)` |
| `O34 (registered_callback_machine / V2)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O40 (registered_callback_machine / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C0 / `(true && register:16:4 == const:1:4)` | `O31 (registered_callback_machine / op5)` |
| `O34 (registered_callback_machine / V2)` | data pointer | 64 bits | whole value | lower alternative | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O30 (registered_callback_machine / op4)` |
| `O40 (registered_callback_machine / V8)` | data pointer | 64 bits | whole value | upper requirement | none | must | C2 / `(true && register:16:4 == const:1:4)` | `O30 (registered_callback_machine / op4)` |
| `O40 (registered_callback_machine / V8)` | data pointer | 64 bits | whole value | upper requirement | read pointee | must | C2 / `(true && register:16:4 == const:1:4)` | `O30 (registered_callback_machine / op4)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C0 | 0 | yes | F2 | - | B1 | e2 | `==` | O36 (32) | O37 (32) | O27 | may |
| C1 | 0 | yes | F2 | - | B1 | e2 | `==` | O36 (32) | O37 (32) | O27 | may |
| C2 | 0 | yes | F2 | - | B1 | e2 | `==` | O36 (32) | O37 (32) | O27 | may |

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
  O16["F1 / V1"]
  O17["F1 / V2"]
  O18["F1 / V3"]
  O19["F1 / V4"]
  O20["F1 / V5"]
  O21["F1 / V6"]
  O22["F1 / V7"]
  O23["F1 / V8"]
  O24["F1 / V9"]
  O33["F2 / V1"]
  O34["F2 / V2"]
  O35["F2 / V3"]
  O36["F2 / V4"]
  O37["F2 / V5"]
  O40["F2 / V8"]
  O41["F2 / V9"]
  O42["F2 / V10"]
  O40 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O31| O34
  O4 -->|exact bits / exact identity / 0..32 to 0..32 / c- / boundary O0| O3
  O22 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O7| O16
  O23 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O8| O17
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O9| O18
  O16 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O10| O19
  O24 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O12| O20
  O17 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O13| O21
  O36 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O33
  O37 -.->|computed dependency / computed / unspecified to unspecified / c- / boundary O27| O33
  O40 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O34
  O41 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O30| O34
  O42 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O35
  O34 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O31| O35
  O40 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c0 / boundary O31| O34
  O40 -->|address expression / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O34
  O40 -->|subobject / delta +8 bytes / address calculation / unspecified to unspecified / c2 / boundary O30| O34
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +8 bytes | address calculation | O40 | unspecified | O34 | unspecified | 0 | `(true && register:16:4 == const:1:4)` | must | 31 |
| exact bits | exact identity | O4 | [0,32) | O3 | [0,32) | - | `true` | must | 0 |
| exact bits | exact identity | O22 | [0,64) | O16 | [0,64) | - | `true` | must | 7 |
| exact bits | exact identity | O23 | [0,64) | O17 | [0,64) | - | `true` | must | 8 |
| exact bits | exact identity | O24 | [0,64) | O18 | [0,64) | - | `true` | must | 9 |
| exact bits | exact identity | O16 | [0,64) | O19 | [0,64) | - | `true` | must | 10 |
| exact bits | exact identity | O24 | [0,64) | O20 | [0,64) | - | `true` | must | 12 |
| exact bits | exact identity | O17 | [0,64) | O21 | [0,64) | - | `true` | must | 13 |
| computed dependency | computed | O36 | unspecified | O33 | unspecified | - | `true` | may | 27 |
| computed dependency | computed | O37 | unspecified | O33 | unspecified | - | `true` | may | 27 |
| computed dependency | address calculation | O40 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | address calculation | O41 | unspecified | O34 | unspecified | - | `true` | may | 30 |
| computed dependency | memory load | O42 | unspecified | O35 | unspecified | - | `true` | may | 31 |
| computed dependency | memory load | O34 | unspecified | O35 | unspecified | - | `true` | may | 31 |
| subobject / delta +8 bytes | address calculation | O40 | unspecified | O34 | unspecified | 0 | `(true && register:16:4 == const:1:4)` | must | 31 |
| address expression / delta +8 bytes | address calculation | O40 | unspecified | O34 | unspecified | 2 | `(true && register:16:4 == const:1:4)` | must | 30 |
| subobject / delta +8 bytes | address calculation | O40 | unspecified | O34 | unspecified | 2 | `(true && register:16:4 == const:1:4)` | must | 30 |

## Independent machine oracle

### MUST

- Both registry calls and the event-dispatch call remain direct opaque external boundaries.
- The callback-local payload LOAD at +0x08 remains guarded by its event == 1 branch.

### MAY

- Either registration may be retained by the opaque registry, but the model does not choose which callback context can reach a future dispatch.

### MUST NOT

- Registration is treated as an immediate call to the callback.
- The registry or dispatch routine is considered fully modeled despite unknown effects.
- The two object contexts are merged into one proven callback receiver.

## Unresolved frontiers

- **call_target_unresolved** at `opaque_event_dispatch_machine/O2`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_unresolved** at `opaque_callback_registry_registration_machine/O5`: The call has an unresolved target alternative; known targets remain indexed separately.
- **call_target_unresolved** at `opaque_callback_registry_registration_machine/O8`: The call has an unresolved target alternative; known targets remain indexed separately.
