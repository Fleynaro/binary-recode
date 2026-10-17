# ContextualPointerCallsiteClassRecovery

A callee's memory use identifies a pointer interpretation that flows across two separate call and return boundaries. The shared formal remains one static node, while actual objects remain callsite-specific alternatives.

## Analysis manifest

| Item | Value |
|---|---|
| Program identity | `contextual-pointer-call-fixture-v1` |
| Model identity | `psm-model-sha256-v14-71ba559a9a8a4533eddf85409c7654f07a553fdc1cfed6e1c3907ee187f09d92` |
| Rule set | `program-semantic-model.rules.v15` |
| Global DFG target epoch | 2 |
| Global DFG machine-data epoch | 0 |
| Completeness | partial |
| Functions / operations / values | 2 / 9 / 15 |
| Memory accesses / transparent queries | 1 / 0 |
| Current memory-state facts | 0 |
| Call input / return queries | 2 / 3 |
| Relations / fields / type uses / frontiers | 38 / 1 / 28 / 1 |
| Source instructions / exact encodings / observed bytes | 2 / 0 / 0 B |
| Source-body ranges / complete function encodings | 0 / 0 |

## Source-body provenance

Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and snapshots retain only digests and address ranges, never raw encodings. A complete-body digest exists only when every in-scope instruction has exactly its declared number of bytes. Mapped ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.

| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |
|---|---:|---:|---|---|---:|
| `repeated_callsite_caller` | 0 / 1 | 0 B | partial | `unavailable` | 0 |
| `pointer_touching_callee` | 0 / 1 | 0 B | partial | `unavailable` | 0 |

## Captured per-function machine profiles

These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` in bytes.

| Function | Memory byte order | ABI calling convention | Machine call effects |
|---|---|---|---|
| `repeated_callsite_caller` at `ram:0x840000` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |
| `pointer_touching_callee` at `ram:0x840100` | unknown | microsoft-x64.windows.v1 (windows)<br/>arguments: 0:integer/pointer@register:0x8:8, 0:floating@register:0x100:8, 1:integer/pointer@register:0x10:8, 1:floating@register:0x108:8, 2:integer/pointer@register:0x40:8, 2:floating@register:0x110:8, 3:integer/pointer@register:0x48:8, 3:floating@register:0x118:8<br/>returns: 0:integer/pointer@register:0x0:8, 0:floating@register:0x100:8, 0:vector@register:0x100:16<br/>preserved: register:0x18:8, register:0x20:8, register:0x28:8, register:0x30:8, register:0x38:8, register:0x60:8, register:0x68:8, register:0x70:8, register:0x78:8, register:0x130:16, register:0x138:16, register:0x140:16, register:0x148:16, register:0x150:16, register:0x158:16, register:0x160:16, register:0x168:16, register:0x170:16, register:0x178:16<br/>shadow: 32 B; first stack argument: +40 B; alignment: 8 B; variadic FP mirror: yes | unknown |

The source sketches below are independent fixture explanations. Only the raw Low P-code and graph records supply machine evidence. Stable node IDs are function-content-qualified in the model even though the report shortens them for readability.

## Function pointer_touching_callee

Entry: `ram:0x840100`; graph revision: 1; operations: 3; values: 6.

### Independent source-model oracle

```c
struct Record { unsigned int value; };
Record *touch_and_return(Record *p) {
    observe(p->value);
    return p;
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x840100 | 0 | INT_ADD | unique:0x840200:8 | register:0x8:8, const:0x10:8 |
| ram:0x840100 | 1 | LOAD | unique:0x840208:4 | const:0x1:8, unique:0x840200:8 |
| ram:0x840100 | 2 | COPY | register:0x0:8 | register:0x8:8 |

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

## Function repeated_callsite_caller

Entry: `ram:0x840000`; graph revision: 2; operations: 6; values: 9.

### Independent source-model oracle

```c
void use_two_records(Record *first, Record *second) {
    Record *a = touch_and_return(first);
    Record *b = touch_and_return(second);
}
```

### Input Low P-code

| Address | P-code ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x840000 | 0 | COPY | register:0x8:8 | register:0x10:8 |
| ram:0x840000 | 1 | CALL | - | const:0x840100:8 |
| ram:0x840000 | 2 | COPY | register:0x18:8 | register:0x0:8 |
| ram:0x840000 | 3 | COPY | register:0x8:8 | register:0x40:8 |
| ram:0x840000 | 4 | CALL | - | const:0x840100:8 |
| ram:0x840000 | 5 | COPY | register:0x48:8 | register:0x0:8 |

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

## Exact value groups

Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does not become bit equality.

| Group | Members |
|---:|---|
| 0 | O6 (F0/V1), O10 (F0/V5) |
| 1 | O7 (F0/V2), O11 (F0/V6) |
| 2 | O8 (F0/V3), O12 (F0/V7) |
| 3 | O9 (F0/V4), O13 (F0/V8) |
| 4 | O20 (F1/V3), O21 (F1/V4) |

## Semantic quantity domains

| Domain | Members | Rules |
|---:|---|---|
| 0 | O6, O10 | `copy.same-width.bits.v1` |
| 1 | O7, O11 | `copy.same-width.bits.v1` |
| 2 | O8, O12 | `copy.same-width.bits.v1` |
| 3 | O9, O13 | `copy.same-width.bits.v1` |
| 4 | O20, O21 | `copy.same-width.bits.v1` |

## Recovered field observations

Content interpretations are machine-use candidates attached to the field's logical value. They do not claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges through extraction and insertion operations. Projected rows are contextual index views of an existing memory observation, not additional LOAD or STORE instructions.

| Owner | Byte offset | Physical width | Logical bits | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |
|---:|---:|---:|---|---|---|---|---|---|---|
| G0 | 16 | 4 bytes | whole access |  | read | unknown (no typed use) | `true` | must | machine observation |

## Observed layout-shape candidates

Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do not prove nominal type identity, allocation identity, or a complete source declaration.

| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | Supporting field rows |
|---:|---|---:|---|---|---|
| S0 | G0 | 1 | yes | +0x10/4B / R | F0 |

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
| G8 | unknown origin | - | - | unknown |
| G9 | unknown origin | - | - | unknown |
| G10 | unknown origin | - | - | unknown |

## Current memory state at access points

Each row describes bytes immediately before the selected field access. Branch predicates in the context column retain historical reachability; the reaching STORE alternatives separately identify the memory epoch and value currently present. A complete row means every modeled path agreed on the current value, while each alternative still preserves its own provenance and route.

| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |
|---:|---|---|---|---|---|---|
| - | No exact current-state fact was established | - | - | - | - | - |

## Type-use evidence

Each row records a machine-supported interpretation use. Pointer rows constrain the address value; they do not claim a pointee type. Context and provenance keep conditional or interprocedural uses separate.

| Subject occurrence | Use | Width | Strength | Context | Provenance occurrence |
|---|---|---:|---|---|---|
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | must | C0 / `true` | `O16 (pointer_touching_callee / op2)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | must | C0 / `true` | `O16 (pointer_touching_callee / op2)` |
| `O14 (repeated_callsite_caller / V9)` | code pointer | unspecified | must | - | `O1 (repeated_callsite_caller / op2)` |
| `O14 (repeated_callsite_caller / V9)` | code pointer | unspecified | must | - | `O4 (repeated_callsite_caller / op5)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | must | C0 / `true` | `O17 (pointer_touching_callee / op3)` |
| `O9 (repeated_callsite_caller / V4)` | data pointer | 64 bits | may | C1 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | `O1 (repeated_callsite_caller / op2)` |
| `O11 (repeated_callsite_caller / V6)` | data pointer | 64 bits | may | C3 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | `O4 (repeated_callsite_caller / op5)` |
| `O6 (repeated_callsite_caller / V1)` | data pointer | 64 bits | may | C2 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | `O1 (repeated_callsite_caller / op2)` |
| `O8 (repeated_callsite_caller / V3)` | data pointer | 64 bits | may | C4 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | `O4 (repeated_callsite_caller / op5)` |
| `O13 (repeated_callsite_caller / V8)` | data pointer | 64 bits | may | C1 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | `O0 (repeated_callsite_caller / op1)` |
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | may | C1 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | `O1 (repeated_callsite_caller / op2)` |
| `O7 (repeated_callsite_caller / V2)` | data pointer | 64 bits | may | C3 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | `O3 (repeated_callsite_caller / op4)` |
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | may | C3 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | `O4 (repeated_callsite_caller / op5)` |
| `O10 (repeated_callsite_caller / V5)` | data pointer | 64 bits | may | C2 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | `O2 (repeated_callsite_caller / op3)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | may | C2 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | `O1 (repeated_callsite_caller / op2)` |
| `O12 (repeated_callsite_caller / V7)` | data pointer | 64 bits | may | C4 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | `O5 (repeated_callsite_caller / op6)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | may | C4 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | `O4 (repeated_callsite_caller / op5)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | may | C0 / `true` | `O16 (pointer_touching_callee / op2)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | may | C1 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | `O17 (pointer_touching_callee / op3)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | may | C3 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | `O17 (pointer_touching_callee / op3)` |
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | may | C2 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | `O17 (pointer_touching_callee / op3)` |
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | may | C4 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | `O17 (pointer_touching_callee / op3)` |
| `O21 (pointer_touching_callee / V4)` | data pointer | 64 bits | may | C0 / `true` | `O16 (pointer_touching_callee / op2)` |
| `O20 (pointer_touching_callee / V3)` | data pointer | 64 bits | may | C0 / `true` | `O17 (pointer_touching_callee / op3)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | may | C1 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | `O15 (pointer_touching_callee / op1)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | may | C2 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | `O15 (pointer_touching_callee / op1)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | may | C3 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | `O15 (pointer_touching_callee / op1)` |
| `O18 (pointer_touching_callee / V1)` | data pointer | 64 bits | may | C4 / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | `O15 (pointer_touching_callee / op1)` |

## Invocation-context field views

Each row keeps the callee's local observation and shows a caller-relative field row only when an exact, unguarded constant address adjustment can be composed through that callsite; certainty never exceeds the call binding. Guarded, computed, or ambiguous routes remain unprojected.

| Callee field observation | Caller field view | Call binding | Invocation context |
|---|---|---|---|
| pointer_touching_callee O2 / G0 +0x10 / 4 bytes | — | repeated_callsite_caller O4 -> pointer_touching_callee O4 | C1 / repeated_callsite_caller / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` |
| pointer_touching_callee O2 / G0 +0x10 / 4 bytes | — | repeated_callsite_caller O6 -> pointer_touching_callee O4 | C3 / repeated_callsite_caller / `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` |

## Typed guard atoms

Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program type alternatives.

| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | Left value (bits) | Right value (bits) | Compare op | Certainty |
|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|
| C1 | 0 | yes | F0 | O21 | - | - | No typed atoms | - | - | - | - |
| C2 | 0 | yes | F0 | O6 | - | - | No typed atoms | - | - | - | - |
| C3 | 0 | yes | F0 | O21 | - | - | No typed atoms | - | - | - | - |
| C4 | 0 | yes | F0 | O8 | - | - | No typed atoms | - | - | - | - |

## Context-qualified relation graph

Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or constant-address or byte-relative view mappings, while dashed edges represent computed or less certain relations. Range labels use begin..end shorthand for half-open bit intervals.

```mermaid
flowchart LR
  O6["F0 / V1"]
  O7["F0 / V2"]
  O8["F0 / V3"]
  O9["F0 / V4"]
  O10["F0 / V5"]
  O11["F0 / V6"]
  O12["F0 / V7"]
  O13["F0 / V8"]
  O18["F1 / V1"]
  O19["F1 / V2"]
  O20["F1 / V3"]
  O21["F1 / V4"]
  O22["F1 / V5"]
  O23["F1 / V6"]
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O16| O18
  O13 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O6 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O2| O10
  O7 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O3| O11
  O8 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O5| O12
  O21 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O18
  O22 -.->|computed dependency / address calculation / unspecified to unspecified / c- / boundary O15| O18
  O23 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O19
  O18 -.->|computed dependency / memory load / unspecified to unspecified / c- / boundary O16| O19
  O21 -->|exact bits / exact identity / 0..64 to 0..64 / c- / boundary O17| O20
  O9 -.->|call argument / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O21
  O9 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O21
  O20 -.->|call return / call return transfer / 0..64 to 0..64 / c2 / boundary O1| O6
  O20 -.->|exact bits / call return transfer / 0..64 to 0..64 / c2 / boundary O1| O6
  O11 -.->|call argument / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O21
  O11 -.->|exact bits / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O21
  O20 -.->|call return / call return transfer / 0..64 to 0..64 / c4 / boundary O4| O8
  O20 -.->|exact bits / call return transfer / 0..64 to 0..64 / c4 / boundary O4| O8
  O13 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O0| O9
  O6 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O2| O10
  O7 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O3| O11
  O8 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O5| O12
  O21 -.->|same object / exact identity / 0..64 to 0..64 / c- / boundary O17| O20
  O9 -.->|same object / call argument transfer / 0..64 to 0..64 / c1 / boundary O1| O21
  O20 -.->|same object / call return transfer / 0..64 to 0..64 / c2 / boundary O1| O6
  O11 -.->|same object / call argument transfer / 0..64 to 0..64 / c3 / boundary O4| O21
  O20 -.->|same object / call return transfer / 0..64 to 0..64 / c4 / boundary O4| O8
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O16| O18
  O21 -->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O15| O18
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O18
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O15| O18
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O18
  O21 -.->|address expression / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O18
  O21 -->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c0 / boundary O15| O18
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c1 / boundary O15| O18
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c2 / boundary O15| O18
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c3 / boundary O15| O18
  O21 -.->|subobject / delta +16 bytes / address calculation / unspecified to unspecified / c4 / boundary O15| O18
```

| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary |
|---|---|---:|---|---:|---|---:|---|---|---:|
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 0 | `true` | must | 16 |
| exact bits | exact identity | O13 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| exact bits | exact identity | O6 | [0,64) | O10 | [0,64) | - | `true` | must | 2 |
| exact bits | exact identity | O7 | [0,64) | O11 | [0,64) | - | `true` | must | 3 |
| exact bits | exact identity | O8 | [0,64) | O12 | [0,64) | - | `true` | must | 5 |
| computed dependency | address calculation | O21 | unspecified | O18 | unspecified | - | `true` | may | 15 |
| computed dependency | address calculation | O22 | unspecified | O18 | unspecified | - | `true` | may | 15 |
| computed dependency | memory load | O23 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| computed dependency | memory load | O18 | unspecified | O19 | unspecified | - | `true` | may | 16 |
| exact bits | exact identity | O21 | [0,64) | O20 | [0,64) | - | `true` | must | 17 |
| call argument | call argument transfer | O9 | [0,64) | O21 | [0,64) | 1 | `true` | may | 1 |
| exact bits | call argument transfer | O9 | [0,64) | O21 | [0,64) | 1 | `true` | may | 1 |
| call return | call return transfer | O20 | [0,64) | O6 | [0,64) | 2 | `target(pointer_touching_callee@ram:8651008)` | may | 1 |
| exact bits | call return transfer | O20 | [0,64) | O6 | [0,64) | 2 | `target(pointer_touching_callee@ram:8651008)` | may | 1 |
| call argument | call argument transfer | O11 | [0,64) | O21 | [0,64) | 3 | `true` | may | 4 |
| exact bits | call argument transfer | O11 | [0,64) | O21 | [0,64) | 3 | `true` | may | 4 |
| call return | call return transfer | O20 | [0,64) | O8 | [0,64) | 4 | `target(pointer_touching_callee@ram:8651008)` | may | 4 |
| exact bits | call return transfer | O20 | [0,64) | O8 | [0,64) | 4 | `target(pointer_touching_callee@ram:8651008)` | may | 4 |
| same object | exact identity | O13 | [0,64) | O9 | [0,64) | - | `true` | must | 0 |
| same object | exact identity | O6 | [0,64) | O10 | [0,64) | - | `true` | must | 2 |
| same object | exact identity | O7 | [0,64) | O11 | [0,64) | - | `true` | must | 3 |
| same object | exact identity | O8 | [0,64) | O12 | [0,64) | - | `true` | must | 5 |
| same object | exact identity | O21 | [0,64) | O20 | [0,64) | - | `true` | must | 17 |
| same object | call argument transfer | O9 | [0,64) | O21 | [0,64) | 1 | `true` | may | 1 |
| same object | call return transfer | O20 | [0,64) | O6 | [0,64) | 2 | `target(pointer_touching_callee@ram:8651008)` | may | 1 |
| same object | call argument transfer | O11 | [0,64) | O21 | [0,64) | 3 | `true` | may | 4 |
| same object | call return transfer | O20 | [0,64) | O8 | [0,64) | 4 | `target(pointer_touching_callee@ram:8651008)` | may | 4 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 0 | `true` | must | 16 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 0 | `true` | must | 15 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 1 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | may | 15 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 2 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | may | 15 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 3 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | may | 15 |
| address expression / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 4 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | may | 15 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 0 | `true` | must | 15 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 1 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (true)` | may | 15 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 2 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=2) && (target(pointer_touching_callee@ram:8651008))` | may | 15 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 3 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (true)` | may | 15 |
| subobject / delta +16 bytes | address calculation | O21 | unspecified | O18 | unspecified | 4 | `callsite(psm-function-sha256-v1-6349acd3fe736d0e87c902f8222be601b84048c436ad0a51bc83c811192cf12e,op=5) && (target(pointer_touching_callee@ram:8651008))` | may | 15 |

## Independent machine oracle

### MUST

- Both RCX call inputs and RAX returns have exact, matched same-object routes.
- The callee's field access is retained as a field of its pointer view.

### MAY

- The shared callee formal has two invocation contexts.

### MUST NOT

- The two caller-side object values are not merged into one exact or same-object group.
- A call transfer alone does not prove source-language inheritance.

## Unresolved frontiers

- **storage_is_not_a_return_register** at `repeated_callsite_caller/V2` / context C3 / bits [0,64): Callee return binding includes an unresolved target, clobber, or execution path.
